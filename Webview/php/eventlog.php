<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title> Event Log</title>

</head>
<body>
	<?php include 'menu.php' ?>
	<div class="row">
	  <div class="col-md-6">
	  	<h3>Event Log</h3>

		<table class="table table-hover table-condensed">
			<tr>
				<td width="25%">
					Log Number
				</td>
				<td>
			        <select style="width:120px; height: 36px;"  id="num">
			        	<option value="10">10</option>
			        	<option value="50">50</option>
			        	<option value="100">100</option>
			        	<option value="500">500</option>
			        	<option value="1000">1000</option>
			        	<option value="5000">5000</option>
			        	<option value="all">All</option>
			        </select>
				</td>		

				<td>
					<button id="btn_eventlog_show" class="btn  btn-primary">Export&nbsp;&nbsp;<i class='glyphicon glyphicon-export'></i></button>
					&nbsp;&nbsp;

					<button id="btn_eventlog_erase" class="btn  btn-danger">Erase&nbsp;&nbsp;<i class='glyphicon glyphicon-erase'></i></button>
				</td>	
			</tr>

			<tr>
				<td width="25%">
					Level
				</td>
				<td>
					<select style="width:120px; height: 36px;"  id="level">
						<option value="0">Assert</option>
						<option value="1">Error</option>
						<option value="2">Warning</option>
						<option value="3">Info</option>
						<option value="4">Debug</option>
						<option value="5">Verbose</option>
			        </select>
				</td>		

				<td>
					<button id="btn_level_set" class="btn  btn-primary">Set</button>
					&nbsp;&nbsp;
					<button id="btn_level_get" class="btn  btn-success">Get</button>
				</td>	
			</tr>

			<tr>
				<td width="25%">
					Enable
				</td>
				<td>
					<select style="width:120px; height: 36px;"  id="enable">
						<option value="1">Enable</option>
						<option value="0">Disable</option>
			        </select>
				</td>		

				<td>
					<button id="btn_enable_set" class="btn  btn-primary">Set</button>
					&nbsp;&nbsp;
					<button id="btn_enable_get" class="btn  btn-success">Get</button>
				</td>	
			</tr>
		</table>

		<br><br>
		<span id="exporting">
			<img src="assets/imgs/upload.gif" width="48">
			&nbsp;&nbsp;
			<span id="operations_status" style="color:blue"></span>
		</span>
		
		<span id="stateinfo" style="color:blue">.</span>

		<br><br>
		<div class="alert alert-info" role="alert" id="hint" style="margin-left: 0px;">
			 <strong>Hint <i class="glyphicon glyphicon-exclamation-sign"></i> </strong> <br> <br>
			 <p>1. Do NOT perform other operations during the Export/Erase operations.</p>
			 <p>2. See the 'Debug GUI Starter' window for detailed output info.</p>
		</div>
	  </div>


	</div>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">


    function btn_level_get()
    {
		console.log("btn_level_get...");
		url = "cgi/cgi_dlfiles.php?opt=btn_level_get";
		$.get(url, function(data, status){
			console.log(data);
			$('#level').val( data ).prop('selected',true);
		});
    }

    function btn_enable_get()
    {
		console.log("btn_enable_get...");
		url = "cgi/cgi_dlfiles.php?opt=btn_enable_get";
		$.get(url, function(data, status){
			console.log(data);
			$('#enable').val( data ).prop('selected',true);
		});
    }

	$(document).ready(function(){
		$("#exporting").hide();

		$("#btn_eventlog_show").click(function(){

			if(confirm('The export operation will take some time. Sure? '))
			{
				$("#exporting").show();
				$("#operations_status").html('Exporting, please wait ...');
				$("#stateinfo").html('');

		        url = "cgi/cgi_dlfiles.php?opt=btn_eventlog_show&num=" + $("#num").val();
		        $.get(url, function(data, status) {
		            $("#exporting").hide();
		            $("#operations_status").html('');
		            
		            console.log(data);

		            if (data == "ok")
		            {
		                $("#stateinfo").html("<font color=green>Successfully exported! The file is saved in  <b>\\A-CFP2-DCO-Chameleon\Release\EventLog\\</b> </font>");
		            }
		            else
		            {
		                $("#stateinfo").html("<font color=red>Error!</font>");
		            }
		        
		        });		

			}
		});


		$("#btn_eventlog_erase").click(function(){
			if(confirm('This will remove all event log. Sure? '))
			{
				$("#exporting").show();
				$("#operations_status").html('Erasing, please wait ...');
				$("#stateinfo").html('');

		        url = "cgi/cgi_dlfiles.php?opt=btn_eventlog_erase";
		        $.get(url, function(data, status) {
		            $("#exporting").hide();
		            $("#operations_status").html('');
		   
		            console.log(data);

		            if (data == "ok")
		            {
		                $("#stateinfo").html("<font color=green>Successfully erased!</font>");
		            }
		            else
		            {
		                $("#stateinfo").html("<font color=red>Error!</font>");
		            }
		        
		        });	
			}
		});



        $("#btn_level_get").click(function(){
            console.log("btn_level_get...");
            btn_level_get();
        });

        $("#btn_level_set").click(function(){
            var level =  $("#level").val();
            console.log("btn_level_set...");
            url = "cgi/cgi_dlfiles.php?opt=btn_level_set" + "&level=" + level;
            $.get(url, function(data, status){
                console.log(data);
            });
        });


        $("#btn_enable_get").click(function(){
            console.log("btn_enable_get...");
            btn_enable_get();
        });

        $("#btn_enable_set").click(function(){
            var enable =  $("#enable").val();
            console.log("btn_enable_set...");
            url = "cgi/cgi_dlfiles.php?opt=btn_enable_set" + "&enable=" + enable;
            $.get(url, function(data, status){
                console.log(data);
            });
        });

		

	});
	</script>
</body>
</html>