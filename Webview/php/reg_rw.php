<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<link href="./assets/toastr.min.css" rel="stylesheet">
	<title>Webview</title>
	<style>

		.reg_field {
		    font-size: 42px;
		    /* font-weight: bolder; */
		    padding-right: 10px;
		    padding-left: 10px;
		    line-height: 64px;
		    width: 180px;
		    border: 1px solid #ccc;
		    height: 54px;
		}

		.prefix{
			font-size:36px;
			line-height:20px;
			color:#ccc;
		}

		.txt{
			width:30px;
			height:30px;
			border: 1px solid #ccc;
			font-size:32;
			font-weight:bolder;
			padding-left:20px;
			background:#eee;
		}

		.idx{
			width:60px;
			height:27px;
			border:10px;
			font-size:12px;
			padding-left:40px;
			padding-top:0px;
			color:#ccc;
		}

		.txt1{
			width:60px;
			height:60px;
			border: 1px solid #ccc;
			font-size:32;
			font-weight:bolder;
			padding:0px;
			margin:0px;
			background:#FFFFFF;
		}


		.hex_ret {
		    width: 280x;
		    display: inline-block;
		    height: 54px;
		    line-height: 54px;
		    border: 1px solid #ccc;
		    font-size: 42px;
		    /* font-weight: bolder; */
		    padding-right: 10px;
		    padding-left: 10px;
		    margin-top: 20px;
		    margin-bottom: 20px;
		    margin-right: 20px;
		    background: #FFFFCC;
		    border-radius: 10px;
		}

		.dec_ret {
		    width: 280x;
		    display: inline-block;
		    height: 54px;
		    line-height: 54px;
		    border: 1px solid #ccc;
		    font-size: 42px;
		    /* font-weight: bolder; */
		    padding-right: 10px;
		    padding-left: 10px;
		    margin-top: 20px;
		    margin-bottom: 20px;
		    margin-right: 20px;
		    background: #FFFFCC;
		    border-radius: 10px;
		}		

		.reg_bit{
			width:60px;
			height:60px;
			border: 1px solid #ccc;
			font-size:32px;
			font-weight:bolder;
			padding-left:20px;
			background:#FFFFFF;
		}

	</style>

	<?php 
		$reg_length = 16;
	?>
</head>

<body>

	<?php include 'menu.php' ?>

<!-- 	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>  -->

	<div class="row">
	

	<div id="myTabs">
		<!-- Nav tabs -->
		<ul class="nav nav-tabs" role="tablist">
			<li role="presentation" class="active"><a href="#bit_rw" aria-controls="bit_rw" role="tab" data-toggle="tab">Register Bits Read/Write</a></li>
			<li role="presentation"><a href="#mdio_rw" aria-controls="mdio_rw" role="tab" data-toggle="tab">Register Read/Write</a></li>
		</ul>

		<!-- Tab panes -->
		<div class="tab-content">
			<!-- power setting begin-->
			<div role="tabpanel" class="tab-pane active" id="bit_rw">
			<div style="margin:30px">

				<span class="prefix">Register Address 0x</span>
				<input type="text" id="reg" class='reg_field' maxlength=4 title="Register Address">
				<hr>
				<span class="prefix">Hex Value</span>
				<span id="hex_ret" class="hex_ret" title="HEX Format">
					0x0000
				</span>
				&nbsp;&nbsp;
				<span class="prefix">Dec Value</span>
				<span id="dec_ret" class="dec_ret" title="DEC Format">
					000000
				</span>
				
				<br>
				<table id="wt"> Bit
					<tr>
						<?php for($i=$reg_length-1; $i>=0 ; $i--) {?>
						<td class="txt1">
						<input id='rt_<?= $i ?>' type="number" min="0" max="1" step="1" class="reg_bit" value="0" maxlength="1">
						</td>
						<?php } ?>
					</tr>

					<tr>
						<?php for($i=$reg_length-1; $i>=0 ; $i--) {?>
						<td class="idx"><?= $i ?></td>
						<?php } ?>
					</tr>
				</table>

				<!-- style="font-size:30px;margin-top:0px;height:75px; width:260px;line-height:50px" -->
				<button id="btn_read" class="btn btn-success btn-lg">Read</button>
				&nbsp;&nbsp;&nbsp;&nbsp;
				<button id="btn_write" class="btn btn-primary btn-lg">Write</button>
			</div>				
			</div>

			<div role="tabpanel" class="tab-pane" id="mdio_rw">
			<div style="margin:30px">
					<table>
						<tr style="height:64px">
						<td width="61%">
						<span class="prefix">Register Address</span> 
						</td>

						<td>
						<span class="prefix">0x</span> 
						<input type="text" id="mdio_reg"  class='reg_field'>
						</td>
						</tr>
						
						<tr style="height:64px">
						<td>
						<span class="prefix">Hex Value</span>
						</td>

						<td>
						<span class="prefix">0x</span> 
						<input type="text" class='reg_field' id="hex_ret1" title="HEX Format" onkeyup="verify_and_convert1()">
						</td>
						</tr>

						<tr style="height:64px">
						<td>
						<span class="prefix">Dec Value</span>
						</td>

						<td>
						&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
						<input type="text" class='reg_field' id="dec_ret1" title="DEC Format" onkeyup="verify_and_convert2()">
						</td>
						</tr>

						<tr style="height:64px">
						<td colspan="3">
						<button id="btn_get_mdio_val" class="btn btn-success btn-lg">Read</button>
						&nbsp;&nbsp;
						<button id="btn_set_mdio_val" class="btn btn-primary btn-lg">Write</button>
						</td>
						</tr>


					</table>
			</div>
			</div>
		</div>
	</div>

<!-- 
		<div class="col-md-12">
			
		<div class="md-4">
			<div style="padding-left:80px; padding-top:30px">


			<br><br>

			</div>
			</div>
		</div> -->

	</div>

	<br><br>


	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/toastr.min.js"></script>	

	<script type="text/javascript">
		var t = Date.parse(new Date());
		function check_connect_status()
		{
			$("#info_bar").hide();
			url = "cgi/cgi_host.php?opt=check_connect_status";
			$.get(url, function(data, status){
				//console.log(data);
				if(data == 'connect_error')
				{
					$("#info_bar_text").html("Please check COM port connectivity ...");
					$("#info_bar").show();
				}

			});
		}

		function hex_verify(my_str)
		{
			var my_pattern = /^([a-fA-F0-9]+)$/;
			return my_pattern.test(my_str);
		}

		function dec_verify(my_str)
		{
			var my_pattern = /^\d+$/;
			return my_pattern.test(my_str);
		}


		function convert_hex2dec(my_str)
		{
			$("#dec_ret1").val( parseInt('0x' + my_str) );
		}

		function convert_dec2hex(my_str)
		{
			$("#hex_ret1").val(parseInt(my_str).toString(16).toUpperCase());
		}

		function verify_and_convert1()
		{
			convert_hex2dec($("#hex_ret1").val());
			$("#hex_ret1").val( $("#hex_ret1").val().toUpperCase() );
		}

		function verify_and_convert2()
		{
			convert_dec2hex($("#dec_ret1").val());
		}

		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();

			$("#reg").keyup(function(){
				//$("input").css("background-color","#FFFFCC");
				reg_val = ($("#reg").val()).toUpperCase();
				$("#reg").val(reg_val);
				//alert(reg_val);

				console.log($("#reg").val().toString()[0]);

				if( parseInt($("#reg").val().toString()[0]) == 8 )
				{
					//disable hight 8 bit
					for(i=15;i>7;i--){
						$("#rt_"+i).attr("disabled", "disabled");
						$("#rt_"+i).attr("style", "color:#ccc");
					}
				}
				else
				{
					for(i=15;i>7;i--){
						$("#rt_"+i).removeAttr("disabled");
						$("#rt_"+i).attr("style", "color:#000");
					}
				}
			});


			$("#btn_write").click(function(){
				console.log("btn_write ...");

				b15 = $("#rt_15").val();
				b14 = $("#rt_14").val();
				b13 = $("#rt_13").val();
				b12 = $("#rt_12").val();
				b11 = $("#rt_11").val();
				b10 = $("#rt_10").val();
				b9 = $("#rt_9").val();
				b8 = $("#rt_8").val();
				b7 = $("#rt_7").val();
				b6 = $("#rt_6").val();
				b5 = $("#rt_5").val();
				b4 = $("#rt_4").val();
				b3 = $("#rt_3").val();
				b2 = $("#rt_2").val();
				b1 = $("#rt_1").val();
				b0 = $("#rt_0").val();
				reg_val = b15 + b14 + b13 + b12 + b11 + b10 + b9 + b8 + b7 + b6 + b5 + b4 + b3 + b2 + b1 + b0;
				url = "cgi/cgi_reg.php?opt=set_regval_one&reg_addr=" + '0x' + reg_addr + "&reg_val=" + reg_val;
				$.get(url, function(data, status){
					console.log(data);
				});

			});


			$("#btn_read").click(function(){
			 	reg_addr = $("#reg").val()
				url = "cgi/cgi_reg.php?opt=get_regval_one&reg_addr=" + '0x' + reg_addr + "&_t=" + t;

				$.get(url, function(data, status){
					console.log(data);
					//console.log(parseInt(data), 16)
					for( i=1; i<=16; i++)
					{
						console.log(data[i]);
						$("#rt_"+ (i-1)).val(data[i]);
					}

					len = data.length,
						dataReverse = '';
						for(var i=len-1;i>=0;i--){
						dataReverse += data.charAt(i);
					}
					console.log(dataReverse)

					//console.log(parseInt(data.replace(/\"/gi, ""), 2));
					dec_ret = parseInt(dataReverse.replace(/\"/gi, ""), 2)
					$("#dec_ret").text(dec_ret);
					$("#hex_ret").text('0x' + dec_ret.toString(16).toUpperCase());
				});
			});

			$("#btn_set_mdio_val").click(function(){

					mdio_reg 	= $("#mdio_reg").val();
					hex_ret1 	= $("#hex_ret1").val();
					dec_ret1 	= $("#dec_ret1").val();

					if (!hex_verify(mdio_reg))
					{
						alert('mdio_reg invalid.');
						$("#mdio_reg").focus();
						return false;
					}

					if (!hex_verify(hex_ret1))
					{
						alert('value invalid.');
						$("#hex_ret1").focus();
						return false;
					}

					if (!dec_verify(dec_ret1))
					{
						alert('value invalid.');
						$("#dec_ret1").focus();
						return false;
					}

					url = "cgi/cgi_ddm.php?opt=btn_set_mdio_val" + "&mdio_reg=" + mdio_reg + "&mdio_val=" + hex_ret1;
					
					$.get(url, function(data, status){
						console.log(data);
						toastr["success"]("Register write ok.");
					});
				});

			$("#btn_get_mdio_val").click(function(){
					mdio_reg 	= $("#mdio_reg").val();


					if (!hex_verify(mdio_reg)) 
					{
						alert('mdio_reg invalid.');
						$("#mdio_reg").focus();
						return false;
					}

					url = "cgi/cgi_ddm.php?opt=btn_get_mdio_val" + "&mdio_reg=" + mdio_reg;
					$.get(url, function(data, status){
						console.log(data);
						$("#hex_ret1").val( parseInt(data).toString(16).toUpperCase() );

						$("#dec_ret1").val( data );
					});
			});	

		});
	</script>

</body>
</html>