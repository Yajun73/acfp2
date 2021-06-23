<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - FW Download</title>
</head>
<body>

	<?php include 'menu.php' ?>



	<span style="font-size:36">FW Upgrade</span>
	<div class="row">
	  <div class="col-md-8">
	  <form>
	    <div class="panel panel-primary <?=$Debug?>">
		  <!-- Default panel contents -->
		  
		  <div class="panel-heading">Package</div>
			<table class="table table-condensed">
				<tr>
					<td width=20%>Main MCU File</td>			
					<td colspan="2">					
						<input type="file" id="mainfile" name="mainfile">
					</td>
				</tr>
				<tr>
					<td width=20%>ABC MCU File</td>			
					<td colspan="2">					
						<input type="file" id="abcfile" name="abcfile" >
					</td>
				</tr>
				
				<tr>
					<td colspan="2">
						<button type="button" id="btn_package" class="btn btn-success">Package</button>
					</td>
					
					
				</tr>
			
				
			</table>	
		  </div>
		  
		<div>
					
		<span id="upload"><img src="assets/imgs/upload.gif" width="48"></span>
		<span id="fileinfo"></span>
					

		<div class="panel panel-primary">
		
		  <div class="panel-heading">Upgrade</div>
		  	<table class="table table-hover table-condensed">
			  <tr>
					<td width=20%>Download File</td>			
					<td colspan="2">					
						<input type="file" id="downloadfile" name="downloadfile" >
					</td>
					
					<td colspan="2">
						<button type="button" id="btn_onekey_upgrade" class="btn btn-success">One Key Upgrade</button>
					</td>				
			  </tr>
			  <tr>
			  		<td>&nbsp;</td>
			  </tr>
			</table>
			<table class="table table-hover table-condensed <?=$Debug?>">
			   <tr>
				
					<td>
						<select id="Upgrade_Steps" style="width:320px; height:30px">
							<option value='Download Start'>Download Start</option>
							<option value='Download'>Download</option>
							<option value='Download Complete'>Download Complete</option>
							<option value='Run A'>Run A</option>
							<option value='Run B'>Run B</option>
							<option value='Commit A'>Commit A</option>
							<option value='Commit B'>Commit B</option>
						</select>	
					</td>
					<td colspan="2">
						<button type="button" id="btn_send" class="btn btn-success">Send</button>
					</td>
				<tr>
				<tr>
					<td width=30%>
						<button type="button" id="btn_Get_Upgrade_Status" class="btn btn-success">Get Command Status</button>		
					</td>
				
					<?php 
						for ($x=0; $x<8; $x++) {
					?>
						<tr colspan=2>
							<td id="<?php echo 'upgrade_status_'. $x ?>">--</td>
							<td id="<?php echo 'upgrade_status_value_'. $x ?>">--</td>
						</tr>
					<?php } ?>
					
					
					
			

				</tr>	
				
					
			</table>
			

		  </div>

		</div>	
		</form>
	  </div>

	  <div class="col-md-4">
	   <textarea id="updateinfo" rows="20" cols="50" style="background-color:#FFFFCC"></textarea>				
	  </div>	
	</div>
	

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
	var t;

    function getUpdateInfo()
	{
		// url = "up_info.txt";

		// //Jump to the last line
		// // var d = document.getElementById("updateinfo").scrollHeight;
		// // document.getElementById("updateinfo").scrollTop = d;

		// $.get(url, function(data, status){
		// 	//console.log(data);
		// 	console.log(data);
		// 	$("#updateinfo", document).append(data  + "\r\n");

		// 	//Jump to the last line
		// 	// var d = document.getElementById("updateinfo").scrollHeight;
		// 	// document.getElementById("updateinfo").scrollTop = d;
		// });

		$.ajax({ 
			url: "up_info.txt", 
			dataType: "text",
			async: false,
			cache: false,
			success: function(data){
			console.log(data);
			$("#updateinfo", document).append(data  + "\r\n");
     	 }});
		//  console.log("test!");
		//  $("#updateinfo", document).append("test"  + "\r\n");
	}

	function updateInfo() {
		getUpdateInfo();
		t = setTimeout(updateInfo, 1500);
	}

	$(document).ready(function(){
		$("#upload").hide();
		
		$("#btn_package").click(function(){
			console.log("btn_package...");
			if(($("#mainfile").val() == "") || ($("#abcfile").val() == "") || ($("#packagefile").val() == ""))
			{
				//alert("Please select a file first!");
				$("#fileinfo").html("<font color=red>Please select a file first !</font>");
				return false;
			}
			$("#upload").show();
			$("#fileinfo").html("&nbsp;&nbsp;<font color=green>Please wait, packaging ...</font>");

			var formData = new FormData($("form")[0]);
			var formData1 = new FormData($("form")[1]);
			
			$.ajax({
				url: 'cgi/cgi_upgrade.php?opt=Package',
				type: 'POST',
				data: formData,formData1,
				async: true,
				cache: false,
				contentType: false,
				enctype: 'multipart/form-data',
				processData: false,
				success: function (response) {
					//fileinfo = response.split(",")
					// alert(fileinfo[0] + ": " + fileinfo[1]);
					$("#upload").hide();
					//$("#fileinfo").html("File size: " + fileinfo[1] + " Type: " + fileinfo[2]);
					$("#fileinfo").html(response);
					$("#updateinfo", document).append(response  + "\r\n");
					return true;
				}
			});

			return false;

			
		});
		$("#btn_onekey_upgrade").click(function(){
			console.log("btn_onekey_upgrade...");

			$("#upload").show();
			$("#fileinfo").html("&nbsp;&nbsp;<font color=green>Please wait, upgrading ...</font>");

			$("#updateinfo", document).html("");

			$("#updateinfo", document).append("Upgrade Step1: Download Start..\r\n");

			upgrade_steps = 'Download Start'
			url = "cgi/cgi_upgrade.php?opt=" + upgrade_steps;
			$.get(url, function(response, status){
				console.log(response);	
				$("#updateinfo", document).append("               "+upgrade_steps +" " + response  + "\r\n");
				if(response != "Success!")
				{
					$("#upload").hide();
					$("#fileinfo").html(response);
					$("#updateinfo", document).append("Upgrade Failed!" + "\r\n");
					return false;
				}

				$("#updateinfo", document).append("Upgrade Step2: Download..\r\n");
				if($("#downloadfile").val() == "")
				{
					//alert("Please select a file first!");
					$("#fileinfo").html("<font color=red>Please select a download file first !</font>");
					$("#upload").hide();
					$("#fileinfo").html(response);
					$("#updateinfo", document).append("Upgrade Failed!" + "\r\n");
					return false;
				}
				var formData = new FormData($("form")[0]);	
				upgrade_steps = 'Download'
				$.ajax({
					url: 'cgi/cgi_upgrade.php?opt='+upgrade_steps,
					type: 'POST',
					data: formData,
					async: true,
					cache: false,
					contentType: false,
					enctype: 'multipart/form-data',
					processData: false,
					success: function (response) {
						
						$("#updateinfo", document).append("               "+upgrade_steps +" "+ response  + "\r\n");
						if(response != "Success!")
						{
							$("#upload").hide();
							$("#fileinfo").html(response);
							$("#updateinfo", document).append("Upgrade Failed!" + "\r\n");
							return false;
						}
						$("#updateinfo", document).append("Upgrade Step3: Download Complete..\r\n");
						upgrade_steps = 'Download Complete'
						url = "cgi/cgi_upgrade.php?opt=" + upgrade_steps;
						$.get(url, function(response, status){
							$("#updateinfo", document).append("               "+upgrade_steps +" "+ response  + "\r\n");
							if(response != "Success!")
							{
								$("#upload").hide();
								$("#fileinfo").html(response);
								$("#updateinfo", document).append("Upgrade Failed!" + "\r\n");
								
								return false;
							}
							
							
							upgrade_steps = 'Get Current Image';
							url = "cgi/cgi_upgrade.php?opt=" + upgrade_steps;
							var curImage;
							$.get(url, function(response, status){
								$("#updateinfo", document).append("               "+"Read Current Image =  " + response  + "\r\n");
								curImage = response;
								if(curImage == 'ImageA'){
									upgrade_steps = 'Run B'
								}
								else{
									upgrade_steps = 'Run A'	
								}
								$("#updateinfo", document).append("Upgrade Step4: Run..\r\n");
								
								url = "cgi/cgi_upgrade.php?opt=" + upgrade_steps;
								$.get(url, function(response, status){
									$("#updateinfo", document).append("               "+upgrade_steps +" "+ response  + "\r\n");
									if(response != "Success!")
									{
										$("#upload").hide();
										$("#fileinfo").html(response);
										$("#updateinfo", document).append("Upgrade Failed!" + "\r\n");
										return false;
									}

									$("#updateinfo", document).append("Upgrade Step5: Commit..\r\n");
									if(curImage == 'ImageA'){
										upgrade_steps = 'Commit B'
									}
									else{
										upgrade_steps = 'Commit A'	
									}
							
									url = "cgi/cgi_upgrade.php?opt=" + upgrade_steps;
									$.get(url, function(response, status){
										$("#updateinfo", document).append("               "+upgrade_steps +" "+ response  + "\r\n");

										$("#upload").hide();
										$("#fileinfo").html(response);
										if(response != "Success!")
										{
											$("#updateinfo", document).append("Upgrade Failed!" + "\r\n");
										}
										else{
											$("#updateinfo", document).append("Upgrade Success!" + "\r\n");
										}
										
										
										return true;
									})


								})
							})
								
								

						})


					}

				});
						
			})




			


			



			// updateInfo();
			// if($("#downloadfile").val() == "")
			// {
			// 	//alert("Please select a file first!");
			// 	$("#fileinfo").html("<font color=red>Please select a download file first !</font>");
			// 	return false;
			// }
			// $("#upload").show();
			// $("#fileinfo").html("&nbsp;&nbsp;<font color=green>Please wait, upgrading ...</font>");

			// var formData = new FormData($("form")[0]);
			
			
			// $.ajax({
			// 	url: 'cgi/cgi_upgrade.php?opt=Upgrade',
			// 	type: 'POST',
			// 	data: formData,
			// 	async: true,
			// 	cache: false,
			// 	contentType: false,
			// 	enctype: 'multipart/form-data',
			// 	processData: false,
			// 	success: function (response) {
			// 		//fileinfo = response.split(",")
			// 		// alert(fileinfo[0] + ": " + fileinfo[1]);
			// 		$("#upload").hide();
			// 		//$("#fileinfo").html("File size: " + fileinfo[1] + " Type: " + fileinfo[2]);
			// 		$("#fileinfo").html(response);
			// 		clearTimeout(t);
			// 		return true;
			// 	}
			// });

			return false;

			
		});
		$("#btn_send").click(function(){
			console.log("btn_send...");
			var upgrade_steps = $("#Upgrade_Steps").val();

			if(upgrade_steps == "Download")
			{
				if($("#downloadfile").val() == "")
				{
					//alert("Please select a file first!");
					$("#fileinfo").html("<font color=red>Please select a download file first !</font>");
					return false;
				}
				$("#upload").show();
				$("#fileinfo").html("&nbsp;&nbsp;<font color=green>Please wait, downloading ...</font>");

				var formData = new FormData($("form")[0]);
				
				
				$.ajax({
					url: 'cgi/cgi_upgrade.php?opt=Download',
					type: 'POST',
					data: formData,
					async: true,
					cache: false,
					contentType: false,
					enctype: 'multipart/form-data',
					processData: false,
					success: function (response) {
						//fileinfo = response.split(",")
						// alert(fileinfo[0] + ": " + fileinfo[1]);
						$("#upload").hide();
						//$("#fileinfo").html("File size: " + fileinfo[1] + " Type: " + fileinfo[2]);
						$("#fileinfo").html(response);
						$("#updateinfo", document).append(upgrade_steps + response  + "\r\n");
						return true;
					}
				});


			}
			else
			{
				$("#upload").show();
				$("#fileinfo").html("&nbsp;&nbsp;<font color=green>Please wait ...</font>");
				url = "cgi/cgi_upgrade.php?opt=" + upgrade_steps;
				$.get(url, function(data, status){
					console.log(data);
					$("#upload").hide();
					$("#fileinfo").html(data);
					$("#updateinfo", document).append(upgrade_steps +" " + data  + "\r\n");
				});
			}
			
			
		});
		$("#btn_Get_Upgrade_Status").click(function(){
			console.log("btn_Get_Upgrade_Status...");
			$("#Upgrade_status_info").html("")
			url = "cgi/cgi_upgrade.php?opt=Get Status";
			$.get(url, function(data, status){
				console.log(data);
				d = JSON.parse(data);
				i = 0
				$.each(d,function(index,value){
					console.log(index);
					$("#upgrade_status_"+i).html(index)
					$("#upgrade_status_value_"+i).html(value)
					i = i+1;

				});

			});
		});
		
		
			
		
	
	
	
	
	});

	</script>
</body>
</html>